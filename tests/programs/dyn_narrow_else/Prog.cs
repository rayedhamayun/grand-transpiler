using System;

public class Prog
{
    static string describe(dynamic v)
    {
        if (!(v is int))
        {
            return "not a number";
        }
        else
        {
            return "number " + (v * 2);
        }
    }

    public static void run()
    {
        Console.WriteLine(describe(21));
        Console.WriteLine(describe("21"));
        Console.WriteLine(describe(false));
    }
}
