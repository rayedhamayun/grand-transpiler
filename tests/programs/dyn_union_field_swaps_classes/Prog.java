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

class Circle {
    int r;

    Circle(int r) {
        this.r = r;
    }

    int area() {
        return 3 * r * r;
    }
}

class Holder {
    Object item;

    Holder(Object item) {
        this.item = item;
    }

    String measure() {
        if (item instanceof Circle) {
            return "circle " + ((Circle) item).area();
        }
        return "point " + ((Point) item).sum();
    }
}

public class Prog {
    public static void run() {
        Holder h = new Holder(new Point(1, 2));
        System.out.println(h.measure());
        Circle c = new Circle(2);
        h.item = c;
        System.out.println(h.measure());
        c.r = 3;
        System.out.println(h.measure());
        h.item = new Point(10, 10);
        System.out.println(h.measure());
    }
}
