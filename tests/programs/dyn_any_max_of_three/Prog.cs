using System;

public class Prog
{
    static dynamic max2(dynamic a, dynamic b)
    {
        return a > b ? a : b;
    }

    static dynamic max3(dynamic a, dynamic b, dynamic c)
    {
        return max2(max2(a, b), c);
    }

    public static void run()
    {
        Console.WriteLine(max3(1, 2, 3));
        Console.WriteLine(max3(9, -2, 3));
        Console.WriteLine(max3(-5, -5, -9));
        dynamic m = max3(4, 8, 8);
        Console.WriteLine(m * m);
    }
}
