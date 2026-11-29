using System;

class Settings
{
    public int volume = 5;

    public int louder()
    {
        volume = volume + 1;
        return volume;
    }
}

public class Prog
{
    static dynamic current = null;

    static string volume()
    {
        return current == null ? "unset" : "volume " + current.volume;
    }

    static void init()
    {
        if (current == null)
        {
            current = new Settings();
        }
    }

    public static void run()
    {
        Console.WriteLine(volume());
        init();
        Console.WriteLine(volume());
        current.louder();
        init();
        Console.WriteLine(current.louder());
        Console.WriteLine(volume());
    }
}
