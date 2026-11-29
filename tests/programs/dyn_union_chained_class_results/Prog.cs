using System;

class Square
{
    public int side;

    public Square(int side)
    {
        this.side = side;
    }

    public Square scale(int k)
    {
        return new Square(side * k);
    }

    public int area()
    {
        return side * side;
    }
}

class Rect
{
    public int w;
    public int h;

    public Rect(int w, int h)
    {
        this.w = w;
        this.h = h;
    }

    public Rect scale(int k)
    {
        return new Rect(w * k, h * k);
    }

    public int area()
    {
        return w * h;
    }
}

public class Prog
{
    static int grown(dynamic shape)
    {
        return shape.scale(2).area();
    }

    public static void run()
    {
        dynamic s = new Square(3);
        Console.WriteLine(grown(s));
        s = new Rect(1, 2);
        Console.WriteLine(grown(s));
        Console.WriteLine(grown(new Square(1)) + grown(new Rect(2, 5)));
    }
}
