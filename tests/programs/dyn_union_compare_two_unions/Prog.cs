using System;

public class Prog
{
    static string same(dynamic a, dynamic b)
    {
        return object.Equals(a, b) ? "same" : "differ";
    }

    public static void run()
    {
        dynamic a = 1;
        dynamic b = 1;
        Console.WriteLine(same(a, b));
        b = "1";
        Console.WriteLine(same(a, b));
        a = "1";
        Console.WriteLine(same(a, b));
        a = 2;
        b = 3;
        Console.WriteLine(same(a, b) + " " + same(a + 1, b));
    }
}
