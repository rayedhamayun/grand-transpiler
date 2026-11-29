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
        if (a is int && b is int)
        {
            return "sum " + (a + b);
        }
        if (a is Point && b is int)
        {
            return "shifted " + (a.sum() + b);
        }
        return "mixed";
    }

    public static void run()
    {
        Console.WriteLine(combine(2, 3));
        Console.WriteLine(combine(new Point(1, 1), 10));
        Console.WriteLine(combine("x", new Point(0, 0)));
    }
}
