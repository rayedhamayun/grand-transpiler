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
    static int area(Point p)
    {
        return p.x * p.y;
    }

    public static void run()
    {
        dynamic v = new Point(6, 7);
        Console.WriteLine(area(v));
        Point typed = v;
        Console.WriteLine(typed.sum());
    }
}
