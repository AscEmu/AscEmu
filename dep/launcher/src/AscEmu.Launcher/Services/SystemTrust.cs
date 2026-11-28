using System.ComponentModel;
using System.Diagnostics;
using System.Net;
using System.Net.Security;
using System.Net.Sockets;
using System.Security.Cryptography.X509Certificates;

namespace AscEmu.Launcher.Services;

// Prepares the machine so the client reaches and trusts the logonserver: the portal host maps to the server address in
// the hosts file, and the server's own root certificate (read from its TLS handshake, or a configured file) is trusted
// in the machine root store. Both need elevation, asked once through UAC and only when something is missing.
public static class SystemTrust
{
    public static void Ensure(string host, string serverAddress, int port, string? caPath, Action<string> status)
    {
        if (string.IsNullOrWhiteSpace(serverAddress))
            serverAddress = "127.0.0.1";

        var mapHost = !string.IsNullOrWhiteSpace(host) && !IPAddress.TryParse(host, out _);
        var needHost = mapHost && !IsHostMapped(host) && !Resolves(host);

        var dir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "AscEmu", "Launcher");
        Directory.CreateDirectory(dir);

        // the CA to trust: a configured file, otherwise the root the server presents in its TLS handshake
        string? caFile = null;
        if (!string.IsNullOrEmpty(caPath) && File.Exists(caPath))
        {
            if (!IsTrusted(ThumbprintOfPem(caPath)))
                caFile = caPath;
        }
        else
        {
            var root = CaptureServerRoot(serverAddress, port);
            if (root != null && !IsTrusted(root.Thumbprint))
            {
                caFile = Path.Combine(dir, "server-root.cer");
                File.WriteAllBytes(caFile, root.Export(X509ContentType.Cert));
            }
        }

        if (!needHost && caFile == null)
            return;

        var scriptPath = Path.Combine(dir, "setup-trust.ps1");
        File.WriteAllText(scriptPath, BuildScript(host, serverAddress, caFile, needHost, caFile != null));

        var info = new ProcessStartInfo
        {
            FileName = "powershell.exe",
            Arguments = $"-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File \"{scriptPath}\"",
            UseShellExecute = true,
            Verb = "runas",
            WindowStyle = ProcessWindowStyle.Hidden,
        };

        try
        {
            using var process = Process.Start(info);
            process?.WaitForExit(30000);
            var hostOk = !needHost || IsHostMapped(host);
            var caOk = caFile == null || IsTrusted(ThumbprintOfCer(caFile));
            status(hostOk && caOk ? "Host and certificate prepared" : "Host/certificate setup incomplete");
        }
        catch (Win32Exception)
        {
            status("Host/certificate setup skipped (elevation declined)");
        }
    }

    // connects to the server and returns the root certificate it presents, without validating or trusting anything
    static X509Certificate2? CaptureServerRoot(string serverAddress, int port)
    {
        try
        {
            using var client = new TcpClient();
            if (!client.ConnectAsync(serverAddress, port).Wait(2500))
                return null;

            X509Certificate2? root = null;
            using var tls = new SslStream(client.GetStream(), false, (_, _, chain, _) =>
            {
                if (chain != null && chain.ChainElements.Count > 0)
                    root = new X509Certificate2(chain.ChainElements[^1].Certificate.RawData);
                return true;
            });
            tls.AuthenticateAsClient(serverAddress);
            return root;
        }
        catch
        {
            return null;
        }
    }

    static bool IsTrusted(string? thumbprint)
    {
        if (string.IsNullOrEmpty(thumbprint))
            return false;
        try
        {
            using var store = new X509Store(StoreName.Root, StoreLocation.LocalMachine);
            store.Open(OpenFlags.ReadOnly);
            return store.Certificates.Find(X509FindType.FindByThumbprint, thumbprint, false).Count > 0;
        }
        catch { return false; }
    }

    static string? ThumbprintOfPem(string path)
    {
        try { using var c = X509Certificate2.CreateFromPem(File.ReadAllText(path)); return c.Thumbprint; }
        catch { return null; }
    }

    static string? ThumbprintOfCer(string path)
    {
        try { using var c = new X509Certificate2(path); return c.Thumbprint; }
        catch { return null; }
    }

    static bool Resolves(string host)
    {
        try { return Dns.GetHostAddresses(host).Length > 0; }
        catch { return false; }
    }

    static bool IsHostMapped(string host)
    {
        try
        {
            foreach (var line in File.ReadAllLines(HostsPath))
            {
                var trimmed = line.Trim();
                if (!trimmed.StartsWith('#') && trimmed.Contains(host, StringComparison.OrdinalIgnoreCase))
                    return true;
            }
        }
        catch { }
        return false;
    }

    static string HostsPath => Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.System), "drivers", "etc", "hosts");

    static string BuildScript(string host, string serverAddress, string? caFile, bool addHost, bool addCa)
    {
        var lines = new List<string> { "$ErrorActionPreference = 'Stop'" };
        if (addHost)
        {
            lines.Add("$hosts = \"$env:windir\\System32\\drivers\\etc\\hosts\"");
            lines.Add($"if (-not (Select-String -Path $hosts -Pattern '{host.Replace(".", "\\.")}' -Quiet)) {{ Add-Content -Path $hosts -Value \"`n{serverAddress} {host}\" }}");
        }
        if (addCa && !string.IsNullOrEmpty(caFile))
            lines.Add($"certutil -addstore -f Root \"{caFile}\" | Out-Null");
        return string.Join("\r\n", lines) + "\r\n";
    }
}
