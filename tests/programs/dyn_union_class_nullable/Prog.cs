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
    static string show(dynamic v)
    {
        if (v == null)
        {
            return "nothing";
        }
        if (v is Point)
        {
            return "point " + v.sum();
        }
        return "number " + (v - 1);
    }

    public static void run()
    {
        dynamic slot = null;
        Console.WriteLine(show(slot));
        slot = 10;
        Console.WriteLine(show(slot));
        slot = new Point(3, 3);
        Console.WriteLine(show(slot));
        slot = null;
        Console.WriteLine(show(slot));
    }
}
