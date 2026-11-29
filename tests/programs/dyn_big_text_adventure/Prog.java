class Key {
    String door;

    Key(String door) {
        this.door = door;
    }
}

class Room {
    String name;
    Room north = null;
    Room south = null;
    Room east = null;
    Room west = null;
    Object item = null;
    boolean locked = false;

    Room(String name) {
        this.name = name;
    }
}

class Player {
    Room room;
    int gold = 0;
    Key carrying = null;
    String notes = "";
    int moves = 0;

    Player(Room room) {
        this.room = room;
    }

    String move(String dir) {
        Room next = null;
        if (dir.equals("n")) {
            next = room.north;
        } else if (dir.equals("s")) {
            next = room.south;
        } else if (dir.equals("e")) {
            next = room.east;
        } else if (dir.equals("w")) {
            next = room.west;
        }
        if (next == null) {
            return "you can't go that way";
        }
        if (next.locked) {
            if (carrying != null && carrying.door.equals(next.name)) {
                next.locked = false;
                carrying = null;
            } else {
                return "the " + next.name + " is locked";
            }
        }
        room = next;
        moves++;
        return "you enter the " + next.name;
    }

    String take() {
        Object it = room.item;
        if (it == null) {
            return "nothing here";
        }
        room.item = null;
        if (it instanceof Integer) {
            gold += (Integer) it;
            return "you pick up " + it + " gold";
        }
        if (it instanceof String) {
            notes = notes + "[" + it + "]";
            return "you read: " + it;
        }
        carrying = (Key) it;
        return "you take the key to the " + carrying.door;
    }

    String look() {
        return "you are in the " + room.name + " with " + gold + " gold" + (room.item == null ? "" : "; something is here");
    }
}

class Command {
    String text;
    Command next;

    Command(String text, Command next) {
        this.text = text;
        this.next = next;
    }
}

public class Prog {
    static Command script() {
        Command words = new Command("look", new Command("take", new Command("n", new Command("take", new Command("e", null)))));
        Command last = words;
        while (last.next != null) {
            last = last.next;
        }
        last.next = new Command("s", new Command("e", new Command("take", new Command("w", new Command("n", new Command("e", new Command("take", new Command("look", new Command("x", null)))))))));
        return words;
    }

    public static void run() {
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
        for (Command c = script(); c != null; c = c.next) {
            String result = c.text.equals("take") ? p.take() : c.text.equals("look") ? p.look() : p.move(c.text);
            System.out.println("> " + c.text + ": " + result);
        }
        System.out.println(p.gold + " gold, " + p.moves + " moves, notes " + p.notes);
    }
}
