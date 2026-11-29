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
    static dynamic pick(int k)
    {
        if (k == 0)
        {
            return 7;
        }
        if (k == 1)
        {
            return "seven";
        }
        return new Point(k, 4);
    }

    static string describe(dynamic v)
    {
        if (v is int)
        {
            return "int " + (v * 3);
        }
        if (v is string)
        {
            return "str " + v + "!";
        }
        return "point " + v.sum();
    }

    public static void run()
    {
        for (int k = 0; k < 4; k++)
        {
            Console.WriteLine(describe(pick(k)));
        }
    }
}
