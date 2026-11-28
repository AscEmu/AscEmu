namespace AscEmu.Launcher.Services;

// plain text log of the launcher next to the user settings, started anew once it passes one megabyte
public static class LauncherLog
{
    const long MaximumSize = 1024 * 1024;

    static readonly object Sync = new();
    static readonly string LogPath = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "AscEmu", "Launcher", "launcher.log");
    static bool _opened;

    public static void Write(string text)
    {
        try
        {
            lock (Sync)
            {
                if (!_opened)
                {
                    Directory.CreateDirectory(Path.GetDirectoryName(LogPath)!);
                    if (File.Exists(LogPath) && new FileInfo(LogPath).Length > MaximumSize)
                        File.Delete(LogPath);
                    File.AppendAllText(LogPath, $"{DateTime.Now:yyyy-MM-dd HH:mm:ss.fff} ---- launcher started{Environment.NewLine}");
                    _opened = true;
                }

                File.AppendAllText(LogPath, $"{DateTime.Now:yyyy-MM-dd HH:mm:ss.fff} {text}{Environment.NewLine}");
            }
        }
        catch
        {
        }
    }
}
