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
    static string label(dynamic v)
    {
        if (v is Point)
        {
            return $"({v.x}, {v.y})";
        }
        return $"[{v}]";
    }

    public static void run()
    {
        Console.WriteLine(label(new Point(3, 4)));
        Console.WriteLine(label(8));
        Console.WriteLine(label("eight"));
    }
}
