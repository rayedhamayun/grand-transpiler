using System;

public class Prog
{
    static string describe(dynamic value)
    {
        if (value == null)
        {
            return "nothing";
        }
        return "got " + value;
    }

    public static void run()
    {
        dynamic slot = null;
        Console.WriteLine(describe(slot));
        slot = 12;
        Console.WriteLine(describe(slot));
        slot = "twelve";
        Console.WriteLine(describe(slot));
        slot = null;
        Console.WriteLine(describe(slot));
    }
}
