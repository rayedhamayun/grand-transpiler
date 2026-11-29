using System;

class Shape
{
    public virtual dynamic label()
    {
        return 0;
    }
}

class Square : Shape
{
    public int side;

    public Square(int side)
    {
        this.side = side;
    }

    public override dynamic label()
    {
        return "square " + side;
    }
}

class Dot : Shape
{
    public override dynamic label()
    {
        return 99;
    }
}

public class Prog
{
    static string show(Shape s)
    {
        dynamic l = s.label();
        if (l is int)
        {
            return "#" + (l + 1);
        }
        return "name " + l;
    }

    public static void run()
    {
        Console.WriteLine(show(new Shape()));
        Console.WriteLine(show(new Square(4)));
        Console.WriteLine(show(new Dot()));
    }
}
