using System;

public class Prog
{
    static string big(dynamic v)
    {
        return !(v is int) || v > 100 ? "skip" : "keep " + v;
    }

    public static void run()
    {
        Console.WriteLine(big(7));
        Console.WriteLine(big(700));
        Console.WriteLine(big("x"));
    }
}
