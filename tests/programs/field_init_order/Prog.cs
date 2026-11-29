using System;

class Grid
{
    public int width = 4;
    public int height = 3;
    public int cells;
    public string label;
    public int visits = 0;

    public Grid(int scale)
    {
        cells = width * height;
        label = "grid " + width + "x" + height;
        width = width * scale;
        visits = cells;
    }

    public string describe()
    {
        return label + " now " + width + "x" + height + ", cells " + cells + ", visits " + visits;
    }
}

public class Prog
{
    public static void run()
    {
        Console.WriteLine(new Grid(1).describe());
        Console.WriteLine(new Grid(3).describe());
        Grid g = new Grid(2);
        g.cells = g.width * g.height;
        Console.WriteLine(g.describe());
    }
}
