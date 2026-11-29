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

class Holder
{
    public dynamic item = "empty";

    public string describe()
    {
        if (item is Point)
        {
            return "holds point " + item.sum();
        }
        return "holds " + item;
    }
}

public class Prog
{
    public static void run()
    {
        Holder h = new Holder();
        Console.WriteLine(h.describe());
        h.item = new Point(5, 6);
        Console.WriteLine(h.describe());
        h.item = "note";
        Console.WriteLine(h.describe());
    }
}
