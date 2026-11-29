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
        dynamic p = new Point(3, 9);
        dynamic label = "pt";
        Console.WriteLine($"{label}({p.x}, {p.y}) sums to {p.sum()}");
        p.x = p.x * 2;
        label = label + "2";
        Console.WriteLine($"{label}: {p.x + p.y} and {(p.sum() > 20 ? "big" : "small")}");
    }
}
