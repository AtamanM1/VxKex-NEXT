using System;
using System.Globalization;
using System.IO;
using System.Management.Automation;
using System.Management.Automation.Host;
using System.Management.Automation.Runspaces;
using System.Text;

internal sealed class MammothPowerShellHost : PSHost
{
    private readonly Guid instanceId = Guid.NewGuid();

    public int? ExitCode { get; private set; }

    public override Guid InstanceId { get { return instanceId; } }
    public override string Name { get { return "MammothPowerShellHost"; } }
    public override Version Version { get { return new Version(1, 0); } }
    public override PSHostUserInterface UI { get { return null; } }
    public override CultureInfo CurrentCulture { get { return CultureInfo.CurrentCulture; } }
    public override CultureInfo CurrentUICulture { get { return CultureInfo.CurrentUICulture; } }

    public override void SetShouldExit(int exitCode)
    {
        ExitCode = exitCode;
    }

    public override void EnterNestedPrompt()
    {
        throw new NotSupportedException("Nested PowerShell prompts require an interactive host.");
    }

    public override void ExitNestedPrompt()
    {
        throw new NotSupportedException("Nested PowerShell prompts require an interactive host.");
    }

    public override void NotifyBeginApplication() {}
    public override void NotifyEndApplication() {}

    private static void Forward<T>(PSDataCollection<T> records, TextWriter writer)
    {
        records.DataAdded += delegate(object sender, DataAddedEventArgs args) {
            writer.WriteLine(records[args.Index]);
        };
    }

    public static int Main(string[] args)
    {
        using (var output = TextWriter.Synchronized(
            new StreamWriter(Console.OpenStandardOutput(), new UTF8Encoding(false)) { AutoFlush = true }))
        using (var error = TextWriter.Synchronized(
            new StreamWriter(Console.OpenStandardError(), new UTF8Encoding(false)) { AutoFlush = true }))
        {
            if (args.Length != 1)
            {
                error.WriteLine("Expected one PowerShell script argument.");
                return 2;
            }

            var host = new MammothPowerShellHost();
            try
            {
                using (var runspace = RunspaceFactory.CreateRunspace(host))
                using (var shell = PowerShell.Create())
                using (var input = new PSDataCollection<PSObject>())
                using (var results = new PSDataCollection<PSObject>())
                {
                    runspace.Open();
                    runspace.SessionStateProxy.Path.SetLocation(Environment.CurrentDirectory);
                    shell.Runspace = runspace;
                    shell.AddScript(args[0]);
                    shell.AddCommand("Out-String").AddParameter("Stream");

                    Forward(results, output);
                    Forward(shell.Streams.Information, output);
                    Forward(shell.Streams.Error, error);
                    Forward(shell.Streams.Warning, error);
                    Forward(shell.Streams.Verbose, error);
                    Forward(shell.Streams.Debug, error);

                    input.Complete();
                    shell.EndInvoke(shell.BeginInvoke<PSObject, PSObject>(input, results));
                    return host.ExitCode ?? (shell.HadErrors ? 1 : 0);
                }
            }
            catch (Exception exception)
            {
                if (host.ExitCode.HasValue)
                    return host.ExitCode.Value;

                error.WriteLine(exception);
                return 1;
            }
        }
    }
}
