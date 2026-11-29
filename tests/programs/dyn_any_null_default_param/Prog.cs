using System;

public class Prog
{
    static int scaled(dynamic x, dynamic factor)
    {
        if (x == null)
        {
            x = 10;
        }
        if (factor == null)
        {
            factor = 2;
        }
        return x * factor;
    }

    public static void run()
    {
        Console.WriteLine(scaled(3, 3));
        Console.WriteLine(scaled(null, 3));
        Console.WriteLine(scaled(4, null));
        Console.WriteLine(scaled(null, null));
    }
}
