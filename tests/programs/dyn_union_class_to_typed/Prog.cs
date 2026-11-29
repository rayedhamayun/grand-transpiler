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
    static Point shift(Point p, int by)
    {
        return new Point(p.x + by, p.y + by);
    }

    public static void run()
    {
        dynamic v = 3;
        v = new Point(1, 2);
        if (v is Point)
        {
            Point typed = v;
            Console.WriteLine(shift(typed, 10).sum());
            Console.WriteLine(shift(v, 1).x);
        }
    }
}
