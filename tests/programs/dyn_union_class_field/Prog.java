class Point {
    int x;
    int y;

    Point(int x, int y) {
        this.x = x;
        this.y = y;
    }

    int sum() {
        return x + y;
    }
}

class Holder {
    Object item = "empty";

    String describe() {
        if (item instanceof Point) {
            return "holds point " + ((Point) item).sum();
        }
        return "holds " + item;
    }
}

public class Prog {
    public static void run() {
        Holder h = new Holder();
        System.out.println(h.describe());
        h.item = new Point(5, 6);
        System.out.println(h.describe());
        h.item = "note";
        System.out.println(h.describe());
    }
}
