using System;

public class Prog
{
    static string kind(dynamic v)
    {
        if (v == null)
        {
            return "null";
        }
        if (v is int && v == 0)
        {
            return "zero";
        }
        if (v is string && v == "")
        {
            return "empty";
        }
        return "other " + v;
    }

    public static void run()
    {
        dynamic v = null;
        Console.WriteLine(kind(v));
        v = 0;
        Console.WriteLine(kind(v));
        v = "";
        Console.WriteLine(kind(v));
        v = 4;
        Console.WriteLine(kind(v));
        v = "x";
        Console.WriteLine(kind(v));
    }
}
