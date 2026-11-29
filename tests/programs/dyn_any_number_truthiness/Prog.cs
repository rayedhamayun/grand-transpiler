using System;

public class Prog
{
    static string sign(dynamic v)
    {
        return v != 0 ? (v > 0 ? "positive" : "negative") : "zero";
    }

    public static void run()
    {
        Console.WriteLine(sign(0));
        Console.WriteLine(sign(4));
        Console.WriteLine(sign(-2));
        dynamic n = 3;
        int steps = 0;
        while (n != 0)
        {
            n = n - 1;
            steps++;
        }
        Console.WriteLine(steps + " " + n);
        dynamic left = 0;
        Console.WriteLine(left != 0 ? left : 9);
    }
}
