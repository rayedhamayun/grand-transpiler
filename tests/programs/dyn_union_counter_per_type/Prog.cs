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
        Box list = new Box(3, new Box("ab", new Box(new Point(2, 2), new Box(5, new Box("c", null)))));
        int numbers = 0;
        int total = 0;
        string text = "";
        int points = 0;
        while (list != null)
        {
            dynamic v = list.value;
            if (v is int)
            {
                numbers++;
                total += v;
            }
            else if (v is string)
            {
                text = text + v;
            }
            else
            {
                points += v.sum();
            }
            list = list.next;
        }
        Console.WriteLine(numbers + " " + total);
        Console.WriteLine(text);
        Console.WriteLine(points);
    }
}
