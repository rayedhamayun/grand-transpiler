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
    static string positive(dynamic v)
    {
        return v is Point && v.x > 0 ? "positive point" : "something else";
    }

    public static void run()
    {
        Console.WriteLine(positive(new Point(3, 0)));
        Console.WriteLine(positive(new Point(-3, 0)));
        Console.WriteLine(positive(5));
    }
}
