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
    static string small(dynamic v)
    {
        return !(v is Point) || v.sum() < 5 ? "small" : "large point";
    }

    public static void run()
    {
        Console.WriteLine(small(new Point(1, 1)));
        Console.WriteLine(small(new Point(9, 9)));
        Console.WriteLine(small("text"));
    }
}
