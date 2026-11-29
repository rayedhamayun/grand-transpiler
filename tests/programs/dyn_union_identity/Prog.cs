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
    static string same(dynamic a, dynamic b)
    {
        return object.Equals(a, b) ? "same" : "different";
    }

    public static void run()
    {
        Point p = new Point(1, 1);
        Point q = new Point(1, 1);
        Console.WriteLine(same(p, p));
        Console.WriteLine(same(p, q));
        Console.WriteLine(same(p, 3));
        Console.WriteLine(same(3, 3));
    }
}
