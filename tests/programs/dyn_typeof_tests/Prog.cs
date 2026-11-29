using System;

public class Prog
{
    static string kind(dynamic value)
    {
        if (value is int)
        {
            return "number " + (value + 1);
        }
        if (value is string)
        {
            return "string " + value;
        }
        return "something else";
    }

    public static void run()
    {
        Console.WriteLine(kind(41));
        Console.WriteLine(kind("abc"));
        Console.WriteLine(kind(true));
    }
}
