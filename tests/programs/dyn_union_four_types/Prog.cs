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
    static string kind(dynamic v)
    {
        if (v is bool)
        {
            return v ? "yes" : "no";
        }
        if (v is int)
        {
            return "n" + (v + 1);
        }
        if (v is Point)
        {
            return "p" + v.sum();
        }
        return "s" + v;
    }

    public static void run()
    {
        Console.WriteLine(kind(true));
        Console.WriteLine(kind(false));
        Console.WriteLine(kind(9));
        Console.WriteLine(kind(new Point(4, 5)));
        Console.WriteLine(kind("x"));
    }
}
