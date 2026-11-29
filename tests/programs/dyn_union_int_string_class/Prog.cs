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
    static string describe(dynamic v)
    {
        if (v is Point)
        {
            return "point " + v.sum();
        }
        else if (v is int)
        {
            return "number " + (v * 2);
        }
        else
        {
            return "text " + v;
        }
    }

    public static void run()
    {
        dynamic slot = 4;
        Console.WriteLine(describe(slot));
        slot = "hi";
        Console.WriteLine(describe(slot));
        slot = new Point(2, 3);
        Console.WriteLine(describe(slot));
    }
}
