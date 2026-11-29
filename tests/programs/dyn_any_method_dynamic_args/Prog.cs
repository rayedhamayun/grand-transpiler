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
    public static void run()
    {
        Point p = new Point(1, 1);
        dynamic dx = 2;
        dynamic dy = -1;
        p.x = p.x + dx;
        p.y = p.y + dy;
        Console.WriteLine(p.x + "," + p.y);
        dynamic q = new Point(dx * 3, dy * 3);
        Console.WriteLine(q.sum() + p.sum());
        dx = q.x;
        Console.WriteLine(dx - dy);
    }
}
