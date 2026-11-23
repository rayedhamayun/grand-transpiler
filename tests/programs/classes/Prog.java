class Counter {
    int count = 0;
    String label;
    boolean active = true;

    Counter(String label) {
        this.label = label;
    }

    void add(int amount) {
        count += amount;
        if (count > 10) {
            active = false;
        }
    }

    int next() {
        count++;
        return count;
    }

    String describe() {
        return label + "=" + count + (active ? "" : " (full)");
    }
}

class Pair {
    Counter first;
    Counter second;

    Pair(Counter first, Counter second) {
        this.first = first;
        this.second = second;
    }

    int total() {
        return first.count + second.count;
    }

    Counter larger() {
        return first.count >= second.count ? first : second;
    }
}

class Point {
    int x;
    int y;

    Point move(int dx, int dy) {
        Point moved = new Point();
        moved.x = x + dx;
        moved.y = y + dy;
        return moved;
    }
}

public class Prog {
    static Counter shared = new Counter("shared");

    static void fill(Counter c, int times) {
        for (int i = 0; i < times; i++) {
            c.add(i);
        }
    }

    public static void run() {
        Counter a = new Counter("a");
        Counter b = new Counter("b");
        a.add(3);
        b.next();
        b.next();
        fill(b, 5);
        System.out.println(a.describe());
        System.out.println(b.describe());
        Pair pair = new Pair(a, b);
        System.out.println(pair.total());
        System.out.println(pair.larger().label);
        Counter alias = a;
        alias.add(1);
        System.out.println(a.count);
        System.out.println(alias == a ? "same" : "different");
        System.out.println(a == b ? "same" : "different");
        shared.add(2);
        System.out.println(shared.describe());
        Point p = new Point().move(2, 3).move(1, 1);
        System.out.println(p.x + "," + p.y);
    }
}
