using System;

public class Prog
{
    static string kind(dynamic v)
    {
        return v is int ? "number " + (v - 1)
            : v is string ? "string " + v
            : "bool";
    }

    public static void run()
    {
        Console.WriteLine(kind(10));
        Console.WriteLine(kind("ten"));
        Console.WriteLine(kind(true));
    }
}
