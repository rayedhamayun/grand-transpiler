using System;

public class Prog
{
    static dynamic collatz(dynamic n, dynamic steps)
    {
        if (n == 1)
        {
            return steps;
        }
        if (steps > 15)
        {
            return "long";
        }
        return collatz(n % 2 == 0 ? n / 2 : 3 * n + 1, steps + 1);
    }

    static string report(dynamic v)
    {
        return v is int ? "steps " + v : "gave up (" + v + ")";
    }

    public static void run()
    {
        Console.WriteLine(report(collatz(6, 0)));
        Console.WriteLine(report(collatz(27, 0)));
        Console.WriteLine(report(collatz(1, 0)));
        Console.WriteLine(report(collatz(16, 0)));
    }
}
