class Circle {
    int r;

    Circle(int r) {
        this.r = r;
    }

    int area() {
        return 3 * r * r;
    }

    String name() {
        return "circle";
    }
}

class Square {
    int side;

    Square(int side) {
        this.side = side;
    }

    int area() {
        return side * side;
    }

    String name() {
        return "square";
    }
}

class Triangle {
    int base;
    int height;

    Triangle(int base, int height) {
        this.base = base;
        this.height = height;
    }

    int area() {
        return base * height / 2;
    }

    String name() {
        return "triangle";
    }
}

public class Prog {
    static String describe(Object v) {
        return v instanceof Circle ? "circle r=" + ((Circle) v).r
                : v instanceof Square ? "square s=" + ((Square) v).side
                : "number " + v;
    }

    public static void run() {
        System.out.println(describe(new Circle(4)));
        System.out.println(describe(new Square(9)));
        System.out.println(describe(12));
    }
}
