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

class Registry
{
    public static dynamic last = 0;
    public static int count = 0;

    public static void record(dynamic v)
    {
        Registry.last = v;
        Registry.count++;
    }

    public static string show()
    {
        dynamic v = Registry.last;
        if (v is int)
        {
            return Registry.count + ": number " + v;
        }
        if (v is string)
        {
            return Registry.count + ": string " + v;
        }
        return Registry.count + ": point " + v.sum();
    }
}

public class Prog
{
    public static void run()
    {
        Console.WriteLine(Registry.show());
        Registry.record(5);
        Console.WriteLine(Registry.show());
        Registry.record("five");
        Console.WriteLine(Registry.show());
        Registry.record(new Point(2, 3));
        Console.WriteLine(Registry.show());
    }
}
