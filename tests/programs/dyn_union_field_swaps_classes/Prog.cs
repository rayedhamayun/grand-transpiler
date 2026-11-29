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

class Circle
{
    public int r;

    public Circle(int r)
    {
        this.r = r;
    }

    public int area()
    {
        return 3 * r * r;
    }
}

class Holder
{
    public dynamic item;

    public Holder(dynamic item)
    {
        this.item = item;
    }

    public string measure()
    {
        if (item is Circle)
        {
            return "circle " + item.area();
        }
        return "point " + item.sum();
    }
}

public class Prog
{
    public static void run()
    {
        Holder h = new Holder(new Point(1, 2));
        Console.WriteLine(h.measure());
        h.item = new Circle(2);
        Console.WriteLine(h.measure());
        h.item.r = 3;
        Console.WriteLine(h.measure());
        h.item = new Point(10, 10);
        Console.WriteLine(h.measure());
    }
}
