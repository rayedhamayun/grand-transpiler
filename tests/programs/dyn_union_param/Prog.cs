using System;

public class Prog
{
    static string show(dynamic value)
    {
        return "[" + value + "]";
    }

    public static void run()
    {
        Console.WriteLine(show(7));
        Console.WriteLine(show("seven"));
        Console.WriteLine(show(7) + show("7"));
    }
}
