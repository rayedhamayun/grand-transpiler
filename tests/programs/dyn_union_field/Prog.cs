using System;

class Cell
{
    public dynamic content = 0;

    public void put(dynamic value)
    {
        content = value;
    }

    public string show()
    {
        return "<" + content + ">";
    }
}

public class Prog
{
    public static void run()
    {
        Cell cell = new Cell();
        Console.WriteLine(cell.show());
        cell.put("text");
        Console.WriteLine(cell.show());
        cell.put(42);
        Console.WriteLine(cell.show());
    }
}
