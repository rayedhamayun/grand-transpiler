using System;

public class Prog
{
    static string same(dynamic a, dynamic b)
    {
        return a == b ? "same" : "different";
    }

    public static void run()
    {
        Console.WriteLine(same(1, 1));
        Console.WriteLine(same("x", "x"));
        Console.WriteLine(same(1, 2));
        Console.WriteLine(same("x", "y"));
    }
}
