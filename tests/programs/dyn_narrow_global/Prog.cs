using System;

public class Prog
{
    static dynamic setting = 10;

    static string effective()
    {
        if (setting is int)
        {
            return "level " + (setting + 1);
        }
        return "disabled";
    }

    public static void run()
    {
        Console.WriteLine(effective());
        setting = false;
        Console.WriteLine(effective());
    }
}
