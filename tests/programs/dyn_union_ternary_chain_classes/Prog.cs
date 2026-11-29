using System;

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

    public string name()
    {
        return "circle";
    }
}

class Square
{
    public int side;

    public Square(int side)
    {
        this.side = side;
    }

    public int area()
    {
        return side * side;
    }

    public string name()
    {
        return "square";
    }
}

class Triangle
{
    public int @base;
    public int height;

    public Triangle(int @base, int height)
    {
        this.@base = @base;
        this.height = height;
    }

    public int area()
    {
        return @base * height / 2;
    }

    public string name()
    {
        return "triangle";
    }
}

public class Prog
{
    static string describe(dynamic v)
    {
        return v is Circle ? "circle r=" + v.r
            : v is Square ? "square s=" + v.side
            : "number " + v;
    }

    public static void run()
    {
        Console.WriteLine(describe(new Circle(4)));
        Console.WriteLine(describe(new Square(9)));
        Console.WriteLine(describe(12));
    }
}
