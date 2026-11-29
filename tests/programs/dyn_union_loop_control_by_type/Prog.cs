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
    public dynamic value;
    public Box next;

    public Box(dynamic value, Box next)
    {
        this.value = value;
        this.next = next;
    }
}

public class Prog
{
    public static void run()
    {
        Box list = new Box(1, new Box("skip", new Box(2, new Box(new Point(4, 4), new Box(100, null)))));
        int total = 0;
        int stoppedAt = 0;
        while (list != null)
        {
            dynamic v = list.value;
            list = list.next;
            if (v is string)
            {
                Console.WriteLine("skipping " + v);
                continue;
            }
            if (v is Point)
            {
                stoppedAt = v.sum();
                break;
            }
            total += v;
        }
        Console.WriteLine(total + " " + stoppedAt);
        Console.WriteLine(list == null ? "end" : "stopped early");
    }
}
