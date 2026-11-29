using System;

public class Prog
{
    static int percent(int part, int whole)
    {
        return part * 100 / whole;
    }

    public static int ratio(dynamic done, dynamic total)
    {
        return percent(done, total);
    }

    public static dynamic scaled(dynamic x)
    {
        return x * 4 - 1;
    }

    public static void run()
    {
        Console.WriteLine(percent(1, 4));
    }
}
