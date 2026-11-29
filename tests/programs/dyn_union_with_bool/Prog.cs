using System;

public class Prog
{
    static int weight(dynamic value)
    {
        if (value is bool)
        {
            return value ? 1 : 0;
        }
        if (value is int)
        {
            return value == 0 ? 0 : 2;
        }
        return value == "" ? 0 : 2;
    }

    public static void run()
    {
        dynamic v = true;
        Console.WriteLine(weight(v));
        v = 0;
        Console.WriteLine(weight(v));
        v = "text";
        Console.WriteLine(weight(v));
        v = 5;
        Console.WriteLine(weight(v) + " " + v);
    }
}
