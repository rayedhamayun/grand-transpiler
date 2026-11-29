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
    static dynamic keep(dynamic v)
    {
        return v;
    }

    static dynamic relay(dynamic v)
    {
        return keep(keep(v));
    }

    public static void run()
    {
        dynamic a = relay(new Point(2, 2));
        dynamic b = relay(12);
        Console.WriteLine(a is Point ? "point " + a.sum() : "other");
        Console.WriteLine(b is int ? "number " + (b + 1) : "other");
    }
}
