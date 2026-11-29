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
        if (v == null)
        {
            return "none";
        }
        if (v is Point)
        {
            return "at " + v.x + "/" + v.y;
        }
        return "named " + v + " (" + v.Length + ")";
    }

    public static void run()
    {
        dynamic where = null;
        Console.WriteLine(label(where));
        where = "home";
        Console.WriteLine(label(where));
        where = new Point(4, 2);
        Console.WriteLine(label(where));
        where.y = where.y * 10;
        Console.WriteLine(label(where));
    }
}
