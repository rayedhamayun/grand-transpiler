using System;

class Point
{
    public dynamic x;
    public dynamic y;

    public Point(dynamic x, dynamic y)
    {
        this.x = x;
        this.y = y;
    }

    public dynamic sum()
    {
        return x + y;
    }
}

public class Prog
{
    public static void run()
    {
        Point p = new Point(3, 4);
        Console.WriteLine(p.sum());
        p.x = p.x * 10;
        Console.WriteLine(p.sum());
    }
}
