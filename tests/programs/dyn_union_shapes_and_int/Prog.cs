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
    static int area(dynamic v)
    {
        if (v is Circle)
        {
            return v.area();
        }
        if (v is Square)
        {
            return v.area() + 1;
        }
        return v * v;
    }

    public static void run()
    {
        Console.WriteLine(area(new Circle(2)));
        Console.WriteLine(area(new Square(3)));
        Console.WriteLine(area(5));
    }
}
