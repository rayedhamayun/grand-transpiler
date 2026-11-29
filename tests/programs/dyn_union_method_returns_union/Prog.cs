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

class Parser
{
    public dynamic parse(string text)
    {
        if (text == "origin")
        {
            return new Point(0, 0);
        }
        if (text == "seven")
        {
            return 7;
        }
        return text;
    }
}

public class Prog
{
    public static void run()
    {
        Parser p = new Parser();
        dynamic a = p.parse("origin");
        dynamic b = p.parse("seven");
        dynamic c = p.parse("other");
        Console.WriteLine(a is Point ? "point " + a.sum() : "not a point");
        Console.WriteLine(b is int ? "number " + (b * 3) : "not a number");
        Console.WriteLine(c is string ? "text " + c : "not text");
    }
}
