using System;

public class Prog
{
    static string small(dynamic v)
    {
        if (v is int && v < 10)
        {
            return "small " + v;
        }
        if (v is string && v.Length < 3)
        {
            return "short " + v;
        }
        return "other";
    }

    public static void run()
    {
        dynamic v = 4;
        Console.WriteLine(small(v));
        v = 40;
        Console.WriteLine(small(v));
        v = "ab";
        Console.WriteLine(small(v));
        v = "abcdef";
        Console.WriteLine(small(v));
    }
}
