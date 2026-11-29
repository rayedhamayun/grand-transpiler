class Hero {
    name = "hero";
    hp = 20;
    attack = 5;
    gold = 0;

    alive(): boolean {
        return this.hp > 0;
    }

    tick(game: Game): string {
        let c = game.cells;
        while (c !== null) {
            const e = c.entity;
            if (e instanceof Goblin && e.alive()) {
                e.hp -= this.attack;
                return e.hp > 0 ? "hero hits " + e.name + " (" + e.hp + " left)" : "hero defeats " + e.name;
            }
            c = c.next;
        }
        c = game.cells;
        while (c !== null) {
            const e = c.entity;
            if (e instanceof Chest && !e.opened) {
                e.opened = true;
                this.gold += e.gold;
                return "hero opens the chest: " + e.gold + " gold";
            }
            c = c.next;
        }
        return "hero waits";
    }
}

class Goblin {
    name: string;
    hp: number;
    damage: number;

    constructor(name: string, hp: number, damage: number) {
        this.name = name;
        this.hp = hp;
        this.damage = damage;
    }

    alive(): boolean {
        return this.hp > 0;
    }

    tick(game: Game): string {
        const h = game.hero;
        h.hp -= this.damage;
        return this.name + " hits hero for " + this.damage + " (" + h.hp + " hp)";
    }
}

class Chest {
    gold: number;
    opened = false;

    constructor(gold: number) {
        this.gold = gold;
    }

    alive(): boolean {
        return !this.opened;
    }

    tick(game: Game): string {
        return "";
    }
}

class EntityCell {
    entity: any;
    next: any = null;

    constructor(entity: any) {
        this.entity = entity;
    }
}

class Game {
    hero: Hero;
    cells: any = null;
    tail: any = null;
    turn = 0;

    constructor(hero: Hero) {
        this.hero = hero;
        this.add(hero);
    }

    add(e: any): void {
        const cell = new EntityCell(e);
        if (this.tail === null) {
            this.cells = cell;
        } else {
            this.tail.next = cell;
        }
        this.tail = cell;
    }

    step(): void {
        this.turn++;
        let c = this.cells;
        while (c !== null) {
            const e = c.entity;
            if (e.alive() && this.hero.alive()) {
                const msg = e.tick(this);
                if (msg !== "") {
                    console.log("t" + this.turn + " " + msg);
                }
            }
            c = c.next;
        }
    }
}

export function run(): void {
    const hero = new Hero();
    const game = new Game(hero);
    game.add(new Goblin("grub", 8, 2));
    game.add(new Goblin("snag", 6, 3));
    const chest = new Chest(30);
    game.add(chest);
    while (hero.alive() && !chest.opened && game.turn < 12) {
        game.step();
    }
    console.log("hero " + hero.hp + " hp, " + hero.gold + " gold after " + game.turn + " turns");
}
