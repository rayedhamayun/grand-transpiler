using System;

public class Prog
{
    static dynamic square(dynamic n)
    {
        return n * n;
    }

    static dynamic addAll(dynamic a, dynamic b, dynamic c)
    {
        return a + b + c;
    }

    public static void run()
    {
        Console.WriteLine(square(7));
        Console.WriteLine(addAll(1, 2, 3));
        Console.WriteLine(square(addAll(1, 1, 1)));
    }
}
