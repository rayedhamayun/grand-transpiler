using System;

public class Prog
{
    static dynamic wrap(dynamic text, dynamic edge)
    {
        return edge + text + edge;
    }

    public static void run()
    {
        Console.WriteLine(wrap("core", "*"));
        Console.WriteLine(wrap(wrap("x", "-"), "|"));
    }
}
