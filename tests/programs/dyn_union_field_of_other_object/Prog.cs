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

class Box
{
    public dynamic item = 0;
}

public class Prog
{
    static string inspect(Box box)
    {
        dynamic item = box.item;
        if (item is Point)
        {
            return "box holds point " + item.sum();
        }
        return "box holds " + item;
    }

    public static void run()
    {
        Box box = new Box();
        Console.WriteLine(inspect(box));
        box.item = new Point(4, 4);
        Console.WriteLine(inspect(box));
    }
}
