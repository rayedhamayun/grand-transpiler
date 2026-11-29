class Counter {
    int count = 0;
    int step;

    Counter(int step) {
        this.step = step;
    }

    int tick() {
        count += step;
        return count;
    }
}

class Holder {
    Counter item;

    Holder(Counter item) {
        this.item = item;
    }

    int use() {
        return item.tick();
    }
}

public class Prog {
    public static void run() {
        Holder h = new Holder(new Counter(6));
        h.use();
        System.out.println(h.use());
        System.out.println(h.item.count);
    }
}
