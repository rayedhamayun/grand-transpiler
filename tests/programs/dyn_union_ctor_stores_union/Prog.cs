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

class Wrapper
{
    public dynamic value;

    public Wrapper(dynamic value)
    {
        this.value = value;
    }

    public int weight()
    {
        if (value is Point)
        {
            return value.sum();
        }
        return value;
    }
}

public class Prog
{
    public static void run()
    {
        Console.WriteLine(new Wrapper(new Point(6, 7)).weight());
        Console.WriteLine(new Wrapper(40).weight());
    }
}
