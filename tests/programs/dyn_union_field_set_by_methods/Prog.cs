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

class Cell
{
    public dynamic value = 0;

    public void setText(string t)
    {
        value = t;
    }

    public void setNumber(int n)
    {
        value = n;
    }

    public void setPoint(int x, int y)
    {
        value = new Point(x, y);
    }

    public string show()
    {
        if (value is int)
        {
            return "number " + (value + 1);
        }
        if (value is Point)
        {
            return "point " + value.sum();
        }
        return "text " + value;
    }
}

public class Prog
{
    public static void run()
    {
        Cell c = new Cell();
        Console.WriteLine(c.show());
        c.setText("abc");
        Console.WriteLine(c.show());
        c.setNumber(41);
        Console.WriteLine(c.show());
        c.setPoint(2, 5);
        Console.WriteLine(c.show());
    }
}
