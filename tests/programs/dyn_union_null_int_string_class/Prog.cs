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
        if (v == null)
        {
            return "nothing";
        }
        if (v is int)
        {
            return "number " + (v - 1);
        }
        if (v is Point)
        {
            return "point at " + v.x + "," + v.y;
        }
        return "text " + v;
    }

    public static void run()
    {
        dynamic slot = null;
        Console.WriteLine(describe(slot));
        slot = 10;
        Console.WriteLine(describe(slot));
        slot = new Point(3, 4);
        Console.WriteLine(describe(slot));
        slot = "end";
        Console.WriteLine(describe(slot));
        slot = null;
        Console.WriteLine(describe(slot) + "!");
    }
}
