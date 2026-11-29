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
    static string reset(dynamic v)
    {
        if (v is Point)
        {
            v.x = 10;
            return "point now " + v.sum();
        }
        return "left " + v;
    }

    public static void run()
    {
        Console.WriteLine(reset(new Point(1, 2)));
        Console.WriteLine(reset("text"));
    }
}
