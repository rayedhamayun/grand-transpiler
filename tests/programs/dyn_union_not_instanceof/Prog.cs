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
    static int measure(dynamic v)
    {
        if (!(v is Point))
        {
            return v * 2;
        }
        return v.sum();
    }

    static string label(dynamic v)
    {
        return !(v is Point) ? "plain " + (v + 1) : "point " + v.x;
    }

    public static void run()
    {
        Console.WriteLine(measure(5));
        Console.WriteLine(measure(new Point(3, 4)));
        Console.WriteLine(label(9));
        Console.WriteLine(label(new Point(8, 0)));
    }
}
