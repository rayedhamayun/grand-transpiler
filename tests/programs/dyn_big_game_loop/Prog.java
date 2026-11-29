abstract class Entity {
    abstract boolean alive();

    abstract String tick(Game game);
}

class Hero extends Entity {
    String name = "hero";
    int hp = 20;
    int attack = 5;
    int gold = 0;

    @Override
    boolean alive() {
        return hp > 0;
    }

    @Override
    String tick(Game game) {
        for (EntityCell c = game.cells; c != null; c = c.next) {
            if (c.entity instanceof Goblin && c.entity.alive()) {
                Goblin g = (Goblin) c.entity;
                g.hp -= attack;
                return g.hp > 0 ? "hero hits " + g.name + " (" + g.hp + " left)" : "hero defeats " + g.name;
            }
        }
        for (EntityCell c = game.cells; c != null; c = c.next) {
            if (c.entity instanceof Chest && !((Chest) c.entity).opened) {
                Chest chest = (Chest) c.entity;
                chest.opened = true;
                gold += chest.gold;
                return "hero opens the chest: " + chest.gold + " gold";
            }
        }
        return "hero waits";
    }
}

class Goblin extends Entity {
    String name;
    int hp;
    int damage;

    Goblin(String name, int hp, int damage) {
        this.name = name;
        this.hp = hp;
        this.damage = damage;
    }

    @Override
    boolean alive() {
        return hp > 0;
    }

    @Override
    String tick(Game game) {
        Hero h = game.hero;
        h.hp -= damage;
        return name + " hits hero for " + damage + " (" + h.hp + " hp)";
    }
}

class Chest extends Entity {
    int gold;
    boolean opened = false;

    Chest(int gold) {
        this.gold = gold;
    }

    @Override
    boolean alive() {
        return !opened;
    }

    @Override
    String tick(Game game) {
        return "";
    }
}

class EntityCell {
    Entity entity;
    EntityCell next = null;

    EntityCell(Entity entity) {
        this.entity = entity;
    }
}

class Game {
    Hero hero;
    EntityCell cells = null;
    EntityCell tail = null;
    int turn = 0;

    Game(Hero hero) {
        this.hero = hero;
        add(hero);
    }

    void add(Entity e) {
        EntityCell cell = new EntityCell(e);
        if (tail == null) {
            cells = cell;
        } else {
            tail.next = cell;
        }
        tail = cell;
    }

    void step() {
        turn++;
        for (EntityCell c = cells; c != null; c = c.next) {
            if (c.entity.alive() && hero.alive()) {
                String msg = c.entity.tick(this);
                if (!msg.equals("")) {
                    System.out.println("t" + turn + " " + msg);
                }
            }
        }
    }
}

public class Prog {
    public static void run() {
        Hero hero = new Hero();
        Game game = new Game(hero);
        game.add(new Goblin("grub", 8, 2));
        game.add(new Goblin("snag", 6, 3));
        Chest chest = new Chest(30);
        game.add(chest);
        while (hero.alive() && !chest.opened && game.turn < 12) {
            game.step();
        }
        System.out.println("hero " + hero.hp + " hp, " + hero.gold + " gold after " + game.turn + " turns");
    }
}
