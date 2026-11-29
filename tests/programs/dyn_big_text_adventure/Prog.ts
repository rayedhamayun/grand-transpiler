class Key {
    door: string;

    constructor(door: string) {
        this.door = door;
    }
}

class Room {
    name: string;
    north: any = null;
    south: any = null;
    east: any = null;
    west: any = null;
    item: any = null;
    locked = false;

    constructor(name: string) {
        this.name = name;
    }
}

class Player {
    room: any;
    gold = 0;
    carrying: any = null;
    notes = "";
    moves = 0;

    constructor(room: any) {
        this.room = room;
    }

    move(dir: string): string {
        let next: any = null;
        if (dir === "n") {
            next = this.room.north;
        } else if (dir === "s") {
            next = this.room.south;
        } else if (dir === "e") {
            next = this.room.east;
        } else if (dir === "w") {
            next = this.room.west;
        }
        if (next === null) {
            return "you can't go that way";
        }
        if (next.locked) {
            if (this.carrying !== null && this.carrying.door === next.name) {
                next.locked = false;
                this.carrying = null;
            } else {
                return "the " + next.name + " is locked";
            }
        }
        this.room = next;
        this.moves++;
        return "you enter the " + next.name;
    }

    take(): string {
        const it = this.room.item;
        if (it === null) {
            return "nothing here";
        }
        this.room.item = null;
        if (typeof it === "number") {
            this.gold += it;
            return "you pick up " + it + " gold";
        }
        if (typeof it === "string") {
            this.notes = this.notes + "[" + it + "]";
            return "you read: " + it;
        }
        this.carrying = it;
        return "you take the key to the " + it.door;
    }

    look(): string {
        return "you are in the " + this.room.name + " with " + this.gold + " gold" + (this.room.item === null ? "" : "; something is here");
    }
}

class Command {
    text: string;
    next: Command | null;

    constructor(text: string, next: Command | null) {
        this.text = text;
        this.next = next;
    }
}

function script(): Command {
    const words = new Command("look", new Command("take", new Command("n", new Command("take", new Command("e", null)))));
    let last = words;
    while (last.next !== null) {
        last = last.next;
    }
    last.next = new Command("s", new Command("e", new Command("take", new Command("w", new Command("n", new Command("e", new Command("take", new Command("look", new Command("x", null)))))))));
    return words;
}

export function run(): void {
    const hall = new Room("hall");
    const library = new Room("library");
    const vault = new Room("vault");
    const garden = new Room("garden");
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
    const p = new Player(hall);
    let c: Command | null = script();
    while (c !== null) {
        const result = c.text === "take" ? p.take() : c.text === "look" ? p.look() : p.move(c.text);
        console.log("> " + c.text + ": " + result);
        c = c.next;
    }
    console.log(p.gold + " gold, " + p.moves + " moves, notes " + p.notes);
}
