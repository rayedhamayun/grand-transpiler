using System;

class Key
{
    public string door;

    public Key(string door)
    {
        this.door = door;
    }
}

class Room
{
    public string name;
    public dynamic north = null;
    public dynamic south = null;
    public dynamic east = null;
    public dynamic west = null;
    public dynamic item = null;
    public bool locked = false;

    public Room(string name)
    {
        this.name = name;
    }
}

class Player
{
    public dynamic room;
    public int gold = 0;
    public dynamic carrying = null;
    public string notes = "";
    public int moves = 0;

    public Player(dynamic room)
    {
        this.room = room;
    }

    public string move(string dir)
    {
        dynamic next = null;
        if (dir == "n")
        {
            next = room.north;
        }
        else if (dir == "s")
        {
            next = room.south;
        }
        else if (dir == "e")
        {
            next = room.east;
        }
        else if (dir == "w")
        {
            next = room.west;
        }
        if (next == null)
        {
            return "you can't go that way";
        }
        if (next.locked)
        {
            if (carrying != null && carrying.door == next.name)
            {
                next.locked = false;
                carrying = null;
            }
            else
            {
                return "the " + next.name + " is locked";
            }
        }
        room = next;
        moves++;
        return "you enter the " + next.name;
    }

    public string take()
    {
        dynamic it = room.item;
        if (it == null)
        {
            return "nothing here";
        }
        room.item = null;
        if (it is int)
        {
            gold += it;
            return "you pick up " + it + " gold";
        }
        if (it is string)
        {
            notes = notes + "[" + it + "]";
            return "you read: " + it;
        }
        carrying = it;
        return "you take the key to the " + it.door;
    }

    public string look()
    {
        return "you are in the " + room.name + " with " + gold + " gold" + (room.item == null ? "" : "; something is here");
    }
}

class Command
{
    public string text;
    public Command next;

    public Command(string text, Command next)
    {
        this.text = text;
        this.next = next;
    }
}

public class Prog
{
    static Command script()
    {
        Command words = new Command("look", new Command("take", new Command("n", new Command("take", new Command("e", null)))));
        Command last = words;
        while (last.next != null)
        {
            last = last.next;
        }
        last.next = new Command("s", new Command("e", new Command("take", new Command("w", new Command("n", new Command("e", new Command("take", new Command("look", new Command("x", null)))))))));
        return words;
    }

    public static void run()
    {
        Room hall = new Room("hall");
        Room library = new Room("library");
        Room vault = new Room("vault");
        Room garden = new Room("garden");
        hall.north = library;
        library.south = hall;
        library.east = vault;
        vault.west = library;
        hall.east = garden;
        garden.west = hall;
        hall.item = 10;
        library.item = "the key is in the garden";
        vault.item = 100;
        vault.locked = true;
        garden.item = new Key("vault");
        Player p = new Player(hall);
        Command c = script();
        while (c != null)
        {
            string result = c.text == "take" ? p.take() : c.text == "look" ? p.look() : p.move(c.text);
            Console.WriteLine("> " + c.text + ": " + result);
            c = c.next;
        }
        Console.WriteLine(p.gold + " gold, " + p.moves + " moves, notes " + p.notes);
    }
}
