using System;

class Point
{
    public int x;
    public int y;

    public Point(int x, int y)
    {
        this.x = x;
        this.y = y;
    }

    public int sum()
    {
        return x + y;
    }
}

public class Prog
{
    static string combine(dynamic a, dynamic b)
    {
        if (a is int)
        {
            if (b is int)
            {
                return "nn " + (a + b);
            }
            if (b is Point)
            {
                return "np " + (a * b.sum());
            }
            return "ns " + (a * 2) + b;
        }
        else
        {
            if (b is Point)
            {
                return "sp " + a + b.sum();
            }
            return "ss " + a + b;
        }
    }

    public static void run()
    {
        Console.WriteLine(combine(1, 2));
        Console.WriteLine(combine(3, "x"));
        Console.WriteLine(combine("t", new Point(1, 6)));
        Console.WriteLine(combine("t", "u"));
        Console.WriteLine(combine(4, new Point(2, 3)));
        Console.WriteLine(combine(4, "") == "ns 8" ? "match" : "differs");
    }
}
