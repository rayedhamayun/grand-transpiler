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
    static int size(dynamic v)
    {
        if (v is Point)
        {
            return v.sum();
        }
        if (v is string)
        {
            return 100;
        }
        return v * 2;
    }

    public static void run()
    {
        Console.WriteLine(size(new Point(2, 5)));
        Console.WriteLine(size("abc"));
        Console.WriteLine(size(21));
    }
}
