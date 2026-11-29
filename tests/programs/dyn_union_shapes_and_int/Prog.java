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
    static int area(Object v) {
        if (v instanceof Circle) {
            return ((Circle) v).area();
        }
        if (v instanceof Square) {
            return ((Square) v).area() + 1;
        }
        return (Integer) v * (Integer) v;
    }

    public static void run() {
        System.out.println(area(new Circle(2)));
        System.out.println(area(new Square(3)));
        System.out.println(area(5));
    }
}
