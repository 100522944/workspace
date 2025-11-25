#ifndef RENDER_RAY_INTERSECTION_HPP
#define RENDER_RAY_INTERSECTION_HPP

#include "cylinder.hpp"
#include "material.hpp"
#include "ray.hpp"
#include "scene_descriptor_read.hpp"
#include "sphere.hpp"
#include "vector.hpp"

namespace render {

  // Struct that represents the intersection of a ray with an object
  struct Intersection {
    Vector point;            // intersection point
    Vector normal;           // normal vector in the intersection point
    Material material;       // material of the intersected object
    double t        = 0.0;   // distance from the origin to the ray
    bool front_face = true;  // true if the ray hits the outside surface
  };

  // calculate the discriminant of the quadratic equation ray-sphere
  double obtain_discriminant_Sphere(Ray const & ray, Sphere const & sphere);

  // evaluate the discriminant and returns the distance to the closest point
  // returns t ≥ 0 if there is intersection, -1 if there is no intersection.
  double evaluate_discriminant_Sphere(Ray const & ray, Sphere const & sphere);

  // Calculate the direction vector's orientation of the ray with respect of the normal in the point
  // QUITADO Vector orientation(Vector const & dr, Vector const & dn);

  //  Calculate the ray intersection with the lateral surface of the cylinder. Value of t >0 if
  //  there is an intersection;-1 if there is no intersection
  double cylinder_lateral_intersection(Ray const & ray, Cylinder const & cylinder);

  // Calculate the ray intersection with the base of the cylinder.  upper true for the upper base,
  // false for the inferior.  Value of t >0 if there is an intersection;-1 if there is no
  // intersection
  double cylinder_base_intersection(Ray const & ray, Cylinder const & cylinder, bool upper);

  // returns the normal of the cylinder in a point of its surface
  Vector normal_cylinder(Vector const & point, Cylinder const & cylinder);

  // checks a ray intersection with all the objects of the scene. Returns true if we have an
  // intersection, false if the ray does not collide ray -> ray to proyect scene -> scene that
  // contains the objetcs hit -> reference where we will store the information of the nearest
  // intersection
  bool intersect_scene(Ray const & ray, SceneData const & scene, Intersection & hit);

}  // namespace render

#endif  // RENDER_RAY_INTERSECTION_HPP
