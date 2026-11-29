using System;

class Hero
{
    public string name = "hero";
    public int hp = 20;
    public int attack = 5;
    public int gold = 0;

    public bool alive()
    {
        return hp > 0;
    }

    public string tick(Game game)
    {
        dynamic c = game.cells;
        while (c != null)
        {
            dynamic e = c.entity;
            if (e is Goblin && e.alive())
            {
                e.hp -= attack;
                return e.hp > 0 ? "hero hits " + e.name + " (" + e.hp + " left)" : "hero defeats " + e.name;
            }
            c = c.next;
        }
        c = game.cells;
        while (c != null)
        {
            dynamic e = c.entity;
            if (e is Chest && !e.opened)
            {
                e.opened = true;
                gold += e.gold;
                return "hero opens the chest: " + e.gold + " gold";
            }
            c = c.next;
        }
        return "hero waits";
    }
}

class Goblin
{
    public string name;
    public int hp;
    public int damage;

    public Goblin(string name, int hp, int damage)
    {
        this.name = name;
        this.hp = hp;
        this.damage = damage;
    }

    public bool alive()
    {
        return hp > 0;
    }

    public string tick(Game game)
    {
        Hero h = game.hero;
        h.hp -= damage;
        return name + " hits hero for " + damage + " (" + h.hp + " hp)";
    }
}

class Chest
{
    public int gold;
    public bool opened = false;

    public Chest(int gold)
    {
        this.gold = gold;
    }

    public bool alive()
    {
        return !opened;
    }

    public string tick(Game game)
    {
        return "";
    }
}

class EntityCell
{
    public dynamic entity;
    public dynamic next = null;

    public EntityCell(dynamic entity)
    {
        this.entity = entity;
    }
}

class Game
{
    public Hero hero;
    public dynamic cells = null;
    public dynamic tail = null;
    public int turn = 0;

    public Game(Hero hero)
    {
        this.hero = hero;
        add(hero);
    }

    public void add(dynamic e)
    {
        EntityCell cell = new EntityCell(e);
        if (tail == null)
        {
            cells = cell;
        }
        else
        {
            tail.next = cell;
        }
        tail = cell;
    }

    public void step()
    {
        turn++;
        dynamic c = cells;
        while (c != null)
        {
            dynamic e = c.entity;
            if (e.alive() && hero.alive())
            {
                string msg = e.tick(this);
                if (msg != "")
                {
                    Console.WriteLine("t" + turn + " " + msg);
                }
            }
            c = c.next;
        }
    }
}

public class Prog
{
    public static void run()
    {
        Hero hero = new Hero();
        Game game = new Game(hero);
        game.add(new Goblin("grub", 8, 2));
        game.add(new Goblin("snag", 6, 3));
        Chest chest = new Chest(30);
        game.add(chest);
        while (hero.alive() && !chest.opened && game.turn < 12)
        {
            game.step();
        }
        Console.WriteLine("hero " + hero.hp + " hp, " + hero.gold + " gold after " + game.turn + " turns");
    }
}
