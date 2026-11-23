using System;

abstract class Shape
{
    public static int created = 0;
    protected string label;

    public Shape(string label)
    {
        this.label = label;
        created++;
    }

    public abstract int Area();

    public virtual string Name()
    {
        return "shape";
    }

    public string Describe()
    {
        return label + ": " + Name() + " with area " + Area();
    }
}

class Rect : Shape
{
    public int width;
    public int height;

    public Rect(string label, int width, int height) : base(label)
    {
        this.width = width;
        this.height = height;
    }

    public override int Area() => width * height;

    public override string Name()
    {
        return "rect " + width + "x" + height;
    }
}

class Square : Rect
{
    public Square(string label, int side) : base(label, side, side)
    {
    }

    public override string Name() => "square, a kind of " + base.Name();

    public int Side() => width;
}

class Blob : Shape
{
    public Blob() : base("blob")
    {
    }

    public override int Area() => 7;
}

class Node
{
    public Shape shape;
    public Node next;

    public Node(Shape shape, Node next)
    {
        this.shape = shape;
        this.next = next;
    }
}

public class Prog
{
    static int TotalArea(Node list)
    {
        int total = 0;
        for (Node n = list; n != null; n = n.next)
        {
            total += n.shape.Area();
        }
        return total;
    }

    public static void run()
    {
        Rect r = new Rect("r", 2, 5);
        Square s = new Square("s", 3);
        Shape b = new Blob();
        Node list = new Node(r, new Node(s, new Node(b, null)));
        for (Node n = list; n != null; n = n.next)
        {
            Console.WriteLine(n.shape.Describe());
        }
        Console.WriteLine(TotalArea(list));
        Console.WriteLine(Shape.created);

        int squares = 0;
        int sides = 0;
        for (Node n = list; n != null; n = n.next)
        {
            if (n.shape is Square)
            {
                squares++;
                sides += ((Square)n.shape).Side();
            }
        }
        Console.WriteLine(squares + " " + sides);

        Rect bigger = r.Area() > s.Area() ? r : s;
        Console.WriteLine(bigger.Name());
        Shape same = s;
        Console.WriteLine(same == s ? "same" : "different");
        Console.WriteLine(b is Rect ? "rect" : "not a rect");
    }
}
