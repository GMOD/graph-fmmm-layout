/** \file
 * \brief Declaration of class QuadTreeNodeNM.
 *
 * \author Stefan Hachul
 *
 * \par License:
 * This file is part of the Open Graph Drawing Framework (OGDF).
 *
 * \par
 * Copyright (C)<br>
 * See README.md in the OGDF root directory for details.
 *
 * \par
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * Version 2 or 3 as published by the Free Software Foundation;
 * see the file LICENSE.txt included in the packaging of this file
 * for details.
 *
 * \par
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * \par
 * You should have received a copy of the GNU General Public
 * License along with this program; if not, see
 * http://www.gnu.org/copyleft/gpl.html
 */

#pragma once

#include <ogdf/basic/Graph.h>
#include <ogdf/basic/List.h>
#include <ogdf/basic/geometry.h>
#include <ogdf/energybased/fmmm/new_multipole_method/ParticleInfo.h>

#include <complex>

namespace ogdf {
namespace energybased {
namespace fmmm {

//! Helping data structure that stores the information needed to represent
//! a node of the reduced quad tree in the New Multipole Method (NMM).
class QuadTreeNodeNM {
	//! Outputstream for QuadTreeNodeNM.
	friend std::ostream& operator<<(std::ostream&, const QuadTreeNodeNM&);

	//! Inputstream for QuadTreeNodeNM.
	friend std::istream& operator>>(std::istream&, QuadTreeNodeNM&);

public:
	QuadTreeNodeNM(); //!< constructor
	~QuadTreeNodeNM(); //!< destructor

	void set_Sm_level(int level) { Sm_level = level; }

	void set_Sm_downleftcorner(DPoint dlc) { Sm_downleftcorner = dlc; }

	void set_Sm_boxlength(double len) { Sm_boxlength = len; }

	void set_x_List_ptr(List<ParticleInfo>* x_ptr) { L_x_ptr = x_ptr; }

	void set_y_List_ptr(List<ParticleInfo>* y_ptr) { L_y_ptr = y_ptr; }

	void set_particlenumber_in_subtree(int p) { subtreeparticlenumber = p; }

	void set_Sm_center(std::complex<double> c) { Sm_center = c; }

	void set_contained_nodes(List<node>& list) { contained_nodes = list; }

	//! Where the contained nodes of a leaf start in the particle arrays of NMM
	void set_first_particle(int i) { first_particle = i; }

	void pushBack_contained_nodes(node v) { contained_nodes.pushBack(v); }

	node pop_contained_nodes() { return contained_nodes.popFrontRet(); }

	bool contained_nodes_empty() { return contained_nodes.empty(); }

	void set_I(List<QuadTreeNodeNM*>&& list) { I = std::move(list); }

	void set_D1(List<QuadTreeNodeNM*>&& list) { D1 = std::move(list); }

	void set_D2(List<QuadTreeNodeNM*>&& list) { D2 = std::move(list); }

	void set_M(List<QuadTreeNodeNM*>&& list) { M = std::move(list); }

	//! Reserves space for ME and LE, all coefficients 0
	void init_expansions(int precision) {
		ME = new std::complex<double>[precision + 1]();
		LE = new std::complex<double>[precision + 1]();
	}

	void set_father_ptr(QuadTreeNodeNM* f) { father_ptr = f; }

	void set_child_lt_ptr(QuadTreeNodeNM* c) { child_lt_ptr = c; }

	void set_child_rt_ptr(QuadTreeNodeNM* c) { child_rt_ptr = c; }

	void set_child_lb_ptr(QuadTreeNodeNM* c) { child_lb_ptr = c; }

	void set_child_rb_ptr(QuadTreeNodeNM* c) { child_rb_ptr = c; }

	bool is_root() { return father_ptr == nullptr; }

	bool is_leaf() {
		return child_lt_ptr == nullptr && child_rt_ptr == nullptr && child_lb_ptr == nullptr
				&& child_rb_ptr == nullptr;
	}

	bool child_lt_exists() { return child_lt_ptr != nullptr; }

	bool child_rt_exists() { return child_rt_ptr != nullptr; }

	bool child_lb_exists() { return child_lb_ptr != nullptr; }

	bool child_rb_exists() { return child_rb_ptr != nullptr; }

	int get_Sm_level() const { return Sm_level; }

	DPoint get_Sm_downleftcorner() const { return Sm_downleftcorner; }

	double get_Sm_boxlength() const { return Sm_boxlength; }

	List<ParticleInfo>* get_x_List_ptr() { return L_x_ptr; }

	List<ParticleInfo>* get_y_List_ptr() { return L_y_ptr; }

	int get_particlenumber_in_subtree() const { return subtreeparticlenumber; }

	std::complex<double> get_Sm_center() const { return Sm_center; }

	std::complex<double>* get_local_exp() const { return LE; }

	std::complex<double>* get_multipole_exp() const { return ME; }

	void get_contained_nodes(List<node>& list) const { list = contained_nodes; }

	const List<node>& get_contained_nodes() const { return contained_nodes; }

	int get_first_particle() const { return first_particle; }

	const List<QuadTreeNodeNM*>& get_I() const { return I; }

	const List<QuadTreeNodeNM*>& get_D1() const { return D1; }

	const List<QuadTreeNodeNM*>& get_D2() const { return D2; }

	const List<QuadTreeNodeNM*>& get_M() const { return M; }

	QuadTreeNodeNM* get_father_ptr() const { return father_ptr; }

	QuadTreeNodeNM* get_child_lt_ptr() const { return child_lt_ptr; }

	QuadTreeNodeNM* get_child_rt_ptr() const { return child_rt_ptr; }

	QuadTreeNodeNM* get_child_lb_ptr() const { return child_lb_ptr; }

	QuadTreeNodeNM* get_child_rb_ptr() const { return child_rb_ptr; }

private:
	int Sm_level; //!< level of the small cell
	DPoint Sm_downleftcorner; //!< coords of the down left corner of the small cell
	double Sm_boxlength; //!< length of small cell
	List<ParticleInfo>* L_x_ptr; //!< points to the lists that contain each Particle
	//! of G with its x(y)coordinate in increasing order
	List<ParticleInfo>* L_y_ptr; //!< and a cross reference to the list_item in the
	//! list  with the other coordinate
	int subtreeparticlenumber; //!< the number of particles in the subtree rooted
	//! at this node
	std::complex<double> Sm_center; //!< center of the small cell
	std::complex<double>* ME; //!< Multipole Expansion terms
	std::complex<double>* LE; //!< Locale Expansion terms
	int first_particle = 0; //!< index of the first contained node in NMM's arrays
	List<node> contained_nodes; //!< list of nodes of G that are contained in this
	//! QuadTreeNode  (emty if it is not a leave of
	//! the ModQuadTree
	List<QuadTreeNodeNM*> I; //!< the list of min. ill sep. nodes in DIM2
	List<QuadTreeNodeNM*> D1, D2; //!< list of neighbouring(=D1) and not adjacent(=D2)
	//! leaves for direct force calculation in DIM2
	List<QuadTreeNodeNM*> M; //!< list of nodes with multipole force contribution
	//! like in DIM2
	QuadTreeNodeNM* father_ptr; //!< points to the father node
	QuadTreeNodeNM* child_lt_ptr; //!< points to left top child
	QuadTreeNodeNM* child_rt_ptr; //!< points to right bottom child
	QuadTreeNodeNM* child_lb_ptr; //!< points to left bottom child
	QuadTreeNodeNM* child_rb_ptr; //!< points to right bottom child
};

}
}
}
