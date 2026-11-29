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
    static string check(dynamic v)
    {
        if (v is int)
        {
            return v != 0 ? "truthy" : "falsy";
        }
        if (v is string)
        {
            return v != "" ? "truthy" : "falsy";
        }
        return v != null ? "truthy" : "falsy";
    }

    public static void run()
    {
        Console.WriteLine(check(new Point(0, 0)));
        Console.WriteLine(check(0));
        Console.WriteLine(check(3));
        Console.WriteLine(check(""));
        Console.WriteLine(check("a"));
    }
}
